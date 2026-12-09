---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:27:22 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 31 |
| CPU Cores (end) | 28 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 64 |
| Sample Rate | 1.07/sec |
| Health Score | 67% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 8 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (5 unique values: 28-32 cores)</summary>

```
1796833260 31
1796833265 31
1796833270 29
1796833275 29
1796833280 29
1796833285 29
1796833290 29
1796833295 29
1796833300 29
1796833305 29
1796833310 29
1796833315 29
1796833320 29
1796833325 29
1796833330 32
1796833335 32
1796833340 30
1796833345 30
1796833350 30
1796833356 30
```
</details>

---

