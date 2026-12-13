/* SPDX-FileCopyrightText: 2026 Amalgam Solucoes em TI Ltda. */
/* SPDX-License-Identifier: LGPL-2.1-only */
package com.totalcross.mdb.jvm;

import java.io.File;
import java.io.FileInputStream;
import java.io.FileOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.nio.file.Files;
import java.nio.file.StandardCopyOption;
import java.security.MessageDigest;
import java.security.NoSuchAlgorithmException;
import java.nio.charset.StandardCharsets;
import java.util.Properties;

final class NativeLoader {
    private static final String MANIFEST = "/META-INF/mdb/natives/manifest.properties";
    private static final String FONT_REGULAR_SHA256 = "79e851404657dac2106b3d22ad256d47824a9a5765458edb72c9102a45816d95";
    private static final String FONT_BOLD_SHA256 = "7d0b991ee3e0be7af01ad7ea8cd2beea6c00a25e679a0226b6737f079aafff86";
    private static boolean loaded;
    private static boolean fontRegistered;

    static synchronized void load() {
        if (loaded) return;
        String variant = variant();
        Properties manifest = new Properties();
        try (InputStream input = NativeLoader.class.getResourceAsStream(MANIFEST)) {
            if (input == null) throw new IllegalStateException("MDB native manifest is missing");
            manifest.load(input);
        } catch (IOException error) {
            throw new IllegalStateException("Cannot read MDB native manifest", error);
        }
        String fileName = manifest.getProperty(variant + ".file");
        String expectedHash = manifest.getProperty(variant + ".sha256");
        if (fileName == null || !fileName.matches("[A-Za-z0-9_.-]+") ||
            expectedHash == null || !expectedHash.matches("[0-9a-f]{64}")) {
            throw new UnsupportedOperationException("MDB has no native library for " + variant);
        }
        int dependencyCount;
        try {
            dependencyCount = Integer.parseInt(manifest.getProperty(variant + ".dependencies", "0"));
        } catch (NumberFormatException error) {
            throw new IllegalStateException("Invalid dependency count for " + variant, error);
        }
        if (dependencyCount < 0 || dependencyCount > 8)
            throw new IllegalStateException("Invalid dependency count for " + variant);
        String[] dependencyNames = new String[dependencyCount];
        String[] dependencyHashes = new String[dependencyCount];
        StringBuilder bundleIdentity = new StringBuilder(variant).append('\n').append(expectedHash).append('\n');
        for (int i = 0; i < dependencyCount; i++) {
            String prefix = variant + ".dependency." + i;
            dependencyNames[i] = manifest.getProperty(prefix + ".file");
            dependencyHashes[i] = manifest.getProperty(prefix + ".sha256");
            if (dependencyNames[i] == null || !dependencyNames[i].matches("[A-Za-z0-9_.-]+") ||
                dependencyHashes[i] == null || !dependencyHashes[i].matches("[0-9a-f]{64}"))
                throw new IllegalStateException("Invalid dependency entry " + prefix);
            bundleIdentity.append(dependencyNames[i]).append(':').append(dependencyHashes[i]).append('\n');
        }
        String bundleHash = sha256(bundleIdentity.toString().getBytes(StandardCharsets.UTF_8));
        File directory = new File(new File(new File(System.getProperty("java.io.tmpdir"), "mdb-jni"), variant), bundleHash);
        try {
            if (!directory.isDirectory() && !directory.mkdirs())
                throw new IOException("Cannot create " + directory);
            for (int i = 0; i < dependencyCount; i++) {
                File dependency = extract(variant, dependencyNames[i], dependencyHashes[i], directory);
                System.load(dependency.getAbsolutePath());
            }
            File library = extract(variant, fileName, expectedHash, directory);
            System.load(library.getAbsolutePath());
            directory.setReadable(true, false);
            directory.setWritable(false, false);
            loaded = true;
        } catch (IOException | UnsatisfiedLinkError error) {
            throw new IllegalStateException("Cannot load MDB native library for " + variant, error);
        }
    }

    static synchronized void registerBundledFont() {
        if (fontRegistered) return;
        String variant = variant();
        File directory = new File(new File(new File(System.getProperty("java.io.tmpdir"), "mdb-jni"), variant),
            "fonts-" + FONT_REGULAR_SHA256.substring(0, 16) + "-" + FONT_BOLD_SHA256.substring(0, 16));
        try {
            if (!directory.isDirectory() && !directory.mkdirs())
                throw new IOException("Cannot create " + directory);
            File regular = extractResource("/com/totalcross/mdb/Roboto-Regular.ttf",
                "Roboto-Regular.ttf", FONT_REGULAR_SHA256, directory);
            File bold = extractResource("/com/totalcross/mdb/Roboto-Bold.ttf",
                "Roboto-Bold.ttf", FONT_BOLD_SHA256, directory);
            Class<?> declarations = Class.forName("com.totalcross.mdb.Internal$Native", true,
                                                   MdbRuntime.class.getClassLoader());
            java.lang.reflect.Method register = declarations.getDeclaredMethod("registerFont", String.class);
            register.setAccessible(true);
            Object regularResult = register.invoke(null, regular.getAbsolutePath());
            if (!(regularResult instanceof Integer) || ((Integer)regularResult).intValue() != 0)
                throw new IllegalStateException("MDB bundled Roboto Regular registration failed: " + regularResult);
            Object boldResult = register.invoke(null, bold.getAbsolutePath());
            if (!(boldResult instanceof Integer) || ((Integer)boldResult).intValue() != 0)
                throw new IllegalStateException("MDB bundled Roboto Bold registration failed: " + boldResult);
            directory.setReadable(true, false);
            directory.setWritable(false, false);
            registerDisplayFonts(register, directory.getParentFile());
            fontRegistered = true;
        } catch (ReflectiveOperationException | IOException error) {
            throw new IllegalStateException("Cannot register bundled fonts", error);
        }
    }

    // Only the standalone demo package carries these optional resources.
    // Each physical face is registered as its own family under ABI 2.
    private static void registerDisplayFonts(java.lang.reflect.Method register, File root)
            throws IOException, ReflectiveOperationException {
        String prefix = "/META-INF/mdb/display/";
        if (NativeLoader.class.getResource(prefix + "MDB-Bold.ttf") == null) return;
        String[][] faces = {
            {"MDB-Bold.ttf", "e3dba9b69390b57241d43dcc49df72f07ed151f0ce29c720a851a52d9bc507c0"},
            {"MDB-ExtraBold.ttf", "979f8ed66e5ca0682869e6f19baf282938d5a1da56766afd82ef05533fa63c80"},
            {"MDB-ExtraBoldItalic.ttf", "252e53bdcf4f007da20f83672385f803193a6663a10a2e3925b881aacc40eb5d"}
        };
        for (String[] face : faces) {
            File directory = new File(root, "font-" + face[1].substring(0, 16));
            if (!directory.isDirectory() && !directory.mkdirs() && !directory.isDirectory())
                throw new IOException("Cannot create " + directory);
            File file = extractResource(prefix + face[0], face[0], face[1], directory);
            if (!Integer.valueOf(0).equals(register.invoke(null, file.getAbsolutePath())))
                throw new IllegalStateException("Cannot register " + face[0]);
            directory.setWritable(false, false);
        }
    }

    static String variant() {
        String osName = System.getProperty("os.name", "").toLowerCase();
        String archName = System.getProperty("os.arch", "").toLowerCase();
        String os;
        if (osName.contains("mac") || osName.contains("darwin")) os = "macos";
        else if (osName.contains("win")) os = "windows";
        else if (osName.contains("linux")) os = "linux";
        else throw new UnsupportedOperationException("Unsupported MDB JVM operating system: " + osName);
        String arch;
        if (archName.equals("aarch64") || archName.equals("arm64")) arch = "arm64";
        else if (archName.equals("amd64") || archName.equals("x86_64") || archName.equals("x64")) arch = "x86_64";
        else if (archName.equals("x86") || archName.matches("i[3-6]86")) arch = "x86";
        else throw new UnsupportedOperationException("Unsupported MDB JVM process architecture: " + archName);
        return os + "-" + arch;
    }

    private static String sha256(File file) throws IOException {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            try (InputStream input = new FileInputStream(file)) {
                byte[] buffer = new byte[8192];
                int read;
                while ((read = input.read(buffer)) >= 0) digest.update(buffer, 0, read);
            }
            StringBuilder result = new StringBuilder(64);
            for (byte value : digest.digest()) result.append(String.format("%02x", value & 0xff));
            return result.toString();
        } catch (NoSuchAlgorithmException impossible) {
            throw new AssertionError(impossible);
        }
    }

    private static String sha256(byte[] bytes) {
        try {
            MessageDigest digest = MessageDigest.getInstance("SHA-256");
            byte[] hash = digest.digest(bytes);
            StringBuilder result = new StringBuilder(64);
            for (byte value : hash) result.append(String.format("%02x", value & 0xff));
            return result.toString();
        } catch (NoSuchAlgorithmException impossible) {
            throw new AssertionError(impossible);
        }
    }

    private static File extract(String variant, String fileName, String expectedHash,
                                File directory) throws IOException {
        return extractResource("/META-INF/mdb/natives/" + variant + "/" + fileName,
                               fileName, expectedHash, directory);
    }

    private static File extractResource(String resource, String fileName, String expectedHash,
                                        File directory) throws IOException {
        File destination = new File(directory, fileName);
        if (destination.isFile()) {
            if (!expectedHash.equals(sha256(destination)))
                throw new IOException("Cached MDB native resource has the wrong SHA-256: " + destination);
            return destination;
        }
        File temporary = File.createTempFile("mdb-native-", ".part", directory);
        try (InputStream input = NativeLoader.class.getResourceAsStream(resource);
             FileOutputStream output = new FileOutputStream(temporary)) {
            if (input == null) throw new IOException("Missing resource " + resource);
            byte[] buffer = new byte[8192];
            int read;
            while ((read = input.read(buffer)) >= 0) output.write(buffer, 0, read);
        }
        if (!expectedHash.equals(sha256(temporary))) {
            temporary.delete();
            throw new IOException("SHA-256 mismatch for " + resource);
        }
        try {
            Files.move(temporary.toPath(), destination.toPath(), StandardCopyOption.ATOMIC_MOVE);
        } catch (IOException atomicFailure) {
            if (destination.isFile() && expectedHash.equals(sha256(destination))) temporary.delete();
            else Files.move(temporary.toPath(), destination.toPath(), StandardCopyOption.REPLACE_EXISTING);
        }
        destination.setReadable(true, false);
        destination.setExecutable(true, false);
        destination.setWritable(false, false);
        return destination;
    }
}
