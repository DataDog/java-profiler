---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-18 16:10:59 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 11 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797627923 64
1797627928 64
1797627933 64
1797627938 64
1797627943 64
1797627948 64
1797627953 64
1797627958 64
1797627963 64
1797627968 64
1797627973 64
1797627978 64
1797627983 64
1797627988 64
1797627994 64
1797627999 64
1797628004 64
1797628009 64
1797628014 64
1797628019 64
```
</details>

---

