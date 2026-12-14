/*
 * Copyright 2026, Datadog, Inc.
 * SPDX-License-Identifier: Apache-2.0
 */

package com.datadoghq.profiler;

import java.io.ByteArrayOutputStream;
import java.io.IOException;
import java.io.InputStream;
import java.util.concurrent.atomic.AtomicReference;
import java.util.function.Consumer;

/**
 * Runs tasks inside a compiled frame that HotSpot can deoptimize in place: a caller warmed up with
 * a CHA-devirtualized call, whose dependency a task breaks by loading a second subclass while the
 * caller's frame is on the task thread's stack.
 */
public final class DeoptScenario {
  private final ClassLoader loader;
  private final Consumer<Runnable> caller;

  private DeoptScenario(ClassLoader loader, Consumer<Runnable> caller) {
    this.loader = loader;
    this.caller = caller;
  }

  /**
   * Loads a fresh copy of the caller classes, with an unbroken hierarchy, and runs the caller until
   * the JIT queues it. Compilation runs in the background, so the caller may still be interpreted.
   */
  public static DeoptScenario warmUp() throws ReflectiveOperationException, InterruptedException {
    ClassLoader loader = new DeoptCallerLoader();
    @SuppressWarnings("unchecked")
    Consumer<Runnable> caller =
        (Consumer<Runnable>)
            Class.forName(DeoptCaller.class.getName(), true, loader).getConstructor().newInstance();
    // More task classes than the JIT profiles at task.run(): with fewer, Graal inlines the
    // profiled ones behind a type check and traps on the deopt task before the CHA break.
    Runnable[] tasks = {
      () -> DeoptCaller.sink += 1,
      () -> DeoptCaller.sink += 2,
      () -> DeoptCaller.sink += 3,
      () -> DeoptCaller.sink += 4,
      () -> DeoptCaller.sink += 5,
      () -> DeoptCaller.sink += 6,
      () -> DeoptCaller.sink += 7,
      () -> DeoptCaller.sink += 8,
      () -> DeoptCaller.sink += 9,
      () -> DeoptCaller.sink += 10,
      () -> DeoptCaller.sink += 11,
      () -> DeoptCaller.sink += 12
    };
    for (int i = 0; i < 60_000; i++) {
      caller.accept(tasks[i % tasks.length]);
    }
    Thread.sleep(1000);
    return new DeoptScenario(loader, caller);
  }

  /**
   * Runs task from inside the caller frame on a new thread, waits for it and rethrows its failure.
   */
  public void runInCaller(String threadName, Runnable task) throws InterruptedException {
    Thread worker = new Thread(() -> caller.accept(task), threadName);
    AtomicReference<Throwable> failure = new AtomicReference<>();
    worker.setUncaughtExceptionHandler((t, e) -> failure.set(e));
    worker.start();
    worker.join();
    if (failure.get() != null) {
      throw new AssertionError(threadName + " failed", failure.get());
    }
  }

  /**
   * Loads the second subclass, which breaks the CHA dependency of the compiled caller: HotSpot
   * deoptimizes the caller frames on the stacks in place. Only the first call has an effect.
   */
  public void deoptimizeCaller() {
    try {
      Class.forName(DeoptCaller.class.getName() + "$Circle", true, loader);
    } catch (ClassNotFoundException e) {
      throw new IllegalStateException(e);
    }
  }

  /** Defines its own copy of the DeoptCaller classes, so each copy has an unbroken hierarchy. */
  static final class DeoptCallerLoader extends ClassLoader {
    DeoptCallerLoader() {
      super(DeoptScenario.class.getClassLoader());
    }

    @Override
    protected Class<?> loadClass(String name, boolean resolve) throws ClassNotFoundException {
      String base = DeoptCaller.class.getName();
      if (!name.equals(base) && !name.startsWith(base + "$")) {
        return super.loadClass(name, resolve);
      }
      synchronized (getClassLoadingLock(name)) {
        Class<?> loaded = findLoadedClass(name);
        if (loaded != null) {
          return loaded;
        }
        try (InputStream in = getParent().getResourceAsStream(name.replace('.', '/') + ".class")) {
          if (in == null) {
            throw new ClassNotFoundException(name);
          }
          ByteArrayOutputStream bytes = new ByteArrayOutputStream();
          byte[] buffer = new byte[4096];
          for (int n; (n = in.read(buffer)) > 0; ) {
            bytes.write(buffer, 0, n);
          }
          return defineClass(name, bytes.toByteArray(), 0, bytes.size());
        } catch (IOException e) {
          throw new ClassNotFoundException(name, e);
        }
      }
    }
  }

  /** Calls a task from a frame that the JIT compiles with a CHA-devirtualized call. */
  public static final class DeoptCaller implements Consumer<Runnable> {
    /** Bci of task.run() in call(), between the shape.sides() calls at bci 3 and 17. */
    public static final int RUN_CALL_BCI = 8;

    abstract static class Shape {
      abstract int sides();
    }

    static final class Square extends Shape {
      @Override
      int sides() {
        return 4;
      }
    }

    /** Never referenced: loading it is what invalidates the compiled call(). */
    static final class Circle extends Shape {
      @Override
      int sides() {
        return 0;
      }
    }

    static Shape shape = new Square();
    static volatile int sink;

    @Override
    public void accept(Runnable task) {
      sink += call(task);
    }

    static int call(Runnable task) {
      int before = shape.sides();
      task.run();
      return before + shape.sides();
    }
  }
}
