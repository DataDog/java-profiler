---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-01 14:09:06 EST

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
| CPU Cores (start) | 42 |
| CPU Cores (end) | 42 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 11 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 8 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (3 unique values: 37-47 cores)</summary>

```
1796151952 42
1796151957 42
1796151962 37
1796151967 37
1796151972 37
1796151977 37
1796151982 37
1796151987 37
1796151992 37
1796151997 37
1796152002 37
1796152007 37
1796152012 37
1796152017 42
1796152022 42
1796152027 47
1796152032 47
1796152037 47
1796152042 42
1796152047 42
```
</details>

---

