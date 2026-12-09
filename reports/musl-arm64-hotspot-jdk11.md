---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 13:18:45 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 44 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 9 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 31 |
| Sample Rate | 0.52/sec |
| Health Score | 32% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (2 unique values: 44-64 cores)</summary>

```
1796840013 64
1796840018 64
1796840023 64
1796840028 64
1796840033 64
1796840038 44
1796840043 44
1796840048 44
1796840053 44
1796840058 44
1796840063 44
1796840068 44
1796840073 44
1796840078 44
1796840083 44
1796840088 44
1796840093 44
1796840098 44
1796840103 44
1796840108 44
```
</details>

---

