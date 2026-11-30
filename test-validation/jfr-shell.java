///usr/bin/env jbang "$0" "$@" ; exit $?
//JAVA 25
//DEPS io.btrace:jafar-shell:0.30.0
//DEPS org.slf4j:slf4j-simple:2.0.5
//REPOS mavenCentral

//MAIN io.jafar.shell.Main

/*
 * Copyright 2026, Datadog, Inc.
 *
 * Vendored, version-pinned launcher for jafar-shell (formerly jfr-shell), replacing
 * the jfr-shell@btraceio catalog alias: that alias re-resolves its launcher script
 * from btraceio/jbang-catalog on every fresh CI runner, so its pinned version moves
 * on every upstream release and silently switches versions under CI. Bump the //DEPS
 * pin deliberately, then re-run .gitlab/dd-trace-integration/tests/probe_event_types_real_test.sh.
 *
 * 0.30.0 is verified against the probe and validation scripts on JDK 25 (see
 * PROF-16957): its script engine aborts at the first failed command, so every
 * script invocation that can legitimately fail a `set` (the event-type probe on
 * absent types) must pass `script --continue-on-error` and treat PROBE_COMPLETE
 * in the output, not the exit code, as the completeness signal.
 *
 * CI invokes this through `jbang --java 25`, which overrides the //JAVA directive
 * (upstream marks 0.30.0 //JAVA 26+, but its script/show paths run on 25 and the
 * Tier 3 cells only provision JDK 25 for jbang).
 */
