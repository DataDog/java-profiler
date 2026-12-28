/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler.cpu;

import java.io.OutputStream;
import java.lang.instrument.Instrumentation;
import java.lang.management.ManagementFactory;
import java.net.URL;
import java.net.URLClassLoader;
import java.nio.file.Files;
import java.nio.file.Path;
import java.nio.file.Paths;
import java.util.jar.Attributes;
import java.util.jar.JarOutputStream;
import java.util.jar.Manifest;

/** Exposes the test JVM's {@link Instrumentation} instance at startup or after self-attach. */
public final class RetransformAgent {
  /** The instrumentation instance, or null before the agent is loaded. */
  public static volatile Instrumentation instrumentation;

  private RetransformAgent() {}

  /** Agent entry point for a child JVM launched with {@code -javaagent}. */
  public static void premain(String args, Instrumentation inst) {
    agentmain(args, inst);
  }

  /**
   * Agent entry point for dynamic loading.
   *
   * @param args ignored
   * @param inst the instrumentation instance of this JVM
   */
  public static void agentmain(String args, Instrumentation inst) {
    instrumentation = inst;
  }

  /**
   * Loads this agent into the current JVM through the attach API (by reflection: it lives in
   * jdk.attach, or tools.jar on JDK 8, neither of which the test sources compile against) and
   * returns its {@link Instrumentation}, or null if self-attach is unavailable.
   *
   * @return the instrumentation instance, or null if self-attach is unavailable
   * @throws Exception if attaching or loading the agent fails
   */
  public static Instrumentation load() throws Exception {
    if (instrumentation != null) {
      return instrumentation;
    }
    Class<?> vmClass = attachApi();
    if (vmClass == null) {
      return null;
    }
    Path jar = Files.createTempFile("retransform-agent-", ".jar");
    Manifest manifest = new Manifest();
    Attributes attributes = manifest.getMainAttributes();
    attributes.put(Attributes.Name.MANIFEST_VERSION, "1.0");
    attributes.putValue("Agent-Class", RetransformAgent.class.getName());
    attributes.putValue("Can-Redefine-Classes", "true");
    attributes.putValue("Can-Retransform-Classes", "true");
    try (OutputStream out = Files.newOutputStream(jar);
        JarOutputStream ignored = new JarOutputStream(out, manifest)) {
      // Manifest only: the agent class is loaded from the test classpath.
    }
    String pid = ManagementFactory.getRuntimeMXBean().getName().split("@")[0];
    Object vm = vmClass.getMethod("attach", String.class).invoke(null, pid);
    try {
      vmClass.getMethod("loadAgent", String.class).invoke(vm, jar.toString());
    } finally {
      vmClass.getMethod("detach").invoke(vm);
      Files.deleteIfExists(jar);
    }
    return instrumentation;
  }

  /**
   * Returns {@code com.sun.tools.attach.VirtualMachine}, or null if this JVM has no attach API. On
   * JDK 9+ it comes from the jdk.attach module. On JDK 8 it lives in the JDK's {@code
   * lib/tools.jar}, which isn't on the test classpath, so it is loaded from there with a child
   * class loader; {@code AttachProvider} finds its Linux/macOS provider through the same loader.
   */
  private static Class<?> attachApi() throws Exception {
    try {
      return Class.forName("com.sun.tools.attach.VirtualMachine");
    } catch (ClassNotFoundException e) {
      // JDK 8: java.home is <jdk>/jre
      Path toolsJar =
          Paths.get(System.getProperty("java.home"), "..", "lib", "tools.jar").normalize();
      if (!Files.isRegularFile(toolsJar)) {
        return null;
      }
      ClassLoader loader =
          new URLClassLoader(
              new URL[] {toolsJar.toUri().toURL()}, RetransformAgent.class.getClassLoader());
      return Class.forName("com.sun.tools.attach.VirtualMachine", true, loader);
    }
  }
}
