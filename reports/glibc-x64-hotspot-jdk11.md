---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-10 13:00:25 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 36 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 153 |
| Sample Rate | 2.55/sec |
| Health Score | 159% |
| Threads | 11 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 32 |
| Sample Rate | 0.53/sec |
| Health Score | 33% |
| Threads | 10 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 32-36 cores)</summary>

```
1796925365 36
1796925370 36
1796925375 36
1796925380 36
1796925385 36
1796925390 36
1796925395 36
1796925400 36
1796925406 36
1796925411 34
1796925416 34
1796925421 34
1796925426 34
1796925431 34
1796925436 34
1796925441 34
1796925446 34
1796925451 34
1796925456 34
1796925461 34
```
</details>

---

