---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 06:24:56 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 45 |
| CPU Cores (end) | 56 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 8 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (5 unique values: 43-54 cores)</summary>

```
1796123983 45
1796123988 45
1796123993 45
1796123998 45
1796124003 45
1796124008 43
1796124013 43
1796124018 52
1796124023 52
1796124028 52
1796124033 52
1796124038 52
1796124043 54
1796124048 54
1796124053 54
1796124058 54
1796124063 54
1796124068 54
1796124073 54
1796124078 54
```
</details>

---

