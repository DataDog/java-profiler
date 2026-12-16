---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 05:53:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 73 |
| Sample Rate | 1.22/sec |
| Health Score | 76% |
| Threads | 9 |
| Allocations | 68 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 59-64 cores)</summary>

```
1797418146 59
1797418151 59
1797418156 59
1797418161 59
1797418167 59
1797418172 64
1797418177 64
1797418182 64
1797418187 64
1797418192 64
1797418197 64
1797418202 64
1797418207 64
1797418212 64
1797418217 64
1797418222 64
1797418227 64
1797418232 64
1797418237 64
1797418242 64
```
</details>

---

