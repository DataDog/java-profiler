---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 11:27:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 33 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 65 |
| Sample Rate | 1.08/sec |
| Health Score | 68% |
| Threads | 9 |
| Allocations | 74 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (5 unique values: 28-35 cores)</summary>

```
1796833220 33
1796833225 33
1796833231 33
1796833236 33
1796833241 35
1796833246 35
1796833251 35
1796833256 33
1796833261 33
1796833266 33
1796833271 32
1796833276 32
1796833281 28
1796833286 28
1796833291 28
1796833296 28
1796833301 30
1796833306 30
1796833311 30
1796833316 30
```
</details>

---

