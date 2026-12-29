#!/bin/bash
# Copyright 2026, Datadog, Inc.
set -e
set -x

apt-get update
# Inline chaos builds compile ddprof's debug native library through Gradle.
# Distro packages keep the plot dependencies on Ubuntu's managed Python.
DEBIAN_FRONTEND=noninteractive apt-get install -y wget curl zip unzip time maven jq git \
    build-essential libjemalloc-dev libstdc++6 libtcmalloc-minimal4 python3-numpy python3-matplotlib
rm -rf /var/lib/apt/lists/*

# retrieve the standard benchmark apps
mkdir -p /var/lib/benchmarks
wget -q -O /var/lib/benchmarks/renaissance.jar https://github.com/renaissance-benchmarks/renaissance/releases/download/v0.15.0/renaissance-mit-0.15.0.jar
wget -q -O /var/lib/dacapo.jar https://netix.dl.sourceforge.net/project/dacapobench/9.12-bach-MR1/dacapo-9.12-MR1-bach.jar

