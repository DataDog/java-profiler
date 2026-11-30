///usr/bin/env jbang "$0" "$@" ; exit $?
//JAVA 25
//DEPS io.btrace:jafar-shell:0.29.0
//DEPS org.slf4j:slf4j-simple:2.0.5
//REPOS mavenCentral

//MAIN io.jafar.shell.Main

/*
 * Copyright 2026, Datadog, Inc.
 *
 * Vendored, version-pinned launcher for jafar-shell (formerly jfr-shell), replacing
 * the jfr-shell@btraceio catalog alias: that alias re-resolves its launcher script
 * from btraceio/jbang-catalog on every fresh CI runner, so its pinned version moves
 * on every upstream release and silently switches versions under CI (0.30.0 broke
 * the event-type probe). Bump the //DEPS pin deliberately, then re-run
 * .gitlab/dd-trace-integration/tests/probe_event_types_real_test.sh.
 *
 * CI invokes this through `jbang --java 25`, which overrides the //JAVA directive;
 * 0.29.0 is verified on JDK 25 in the Tier 3 dd-trace-integration cells.
 */
