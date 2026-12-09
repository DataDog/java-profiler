---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 11:27:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 42-64 cores)</summary>

```
1796833251 64
1796833256 64
1796833261 64
1796833266 64
1796833271 64
1796833276 64
1796833281 64
1796833286 64
1796833291 64
1796833296 47
1796833301 47
1796833306 47
1796833311 47
1796833316 47
1796833321 47
1796833326 42
1796833331 42
1796833336 42
1796833341 42
1796833346 42
```
</details>

---

