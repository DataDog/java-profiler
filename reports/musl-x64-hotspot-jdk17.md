---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-08 09:42:28 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 83 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 108 |
| Sample Rate | 1.80/sec |
| Health Score | 112% |
| Threads | 8 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (6 unique values: 61-83 cores)</summary>

```
1796740320 61
1796740325 61
1796740330 61
1796740335 61
1796740340 63
1796740345 63
1796740350 65
1796740355 65
1796740360 65
1796740365 65
1796740370 65
1796740375 65
1796740380 65
1796740385 65
1796740390 65
1796740395 65
1796740400 67
1796740405 67
1796740410 67
1796740415 74
```
</details>

---

