---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 13:18:42 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 37 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 115 |
| Sample Rate | 1.92/sec |
| Health Score | 120% |
| Threads | 10 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 35 |
| Sample Rate | 0.58/sec |
| Health Score | 36% |
| Threads | 10 |
| Allocations | 26 |

<details>
<summary>CPU Timeline (2 unique values: 37-42 cores)</summary>

```
1796840018 37
1796840023 42
1796840028 42
1796840033 42
1796840038 42
1796840043 37
1796840048 37
1796840053 37
1796840058 37
1796840063 37
1796840068 37
1796840073 37
1796840078 37
1796840083 37
1796840088 37
1796840093 37
1796840098 37
1796840103 37
1796840108 37
1796840113 37
```
</details>

---

