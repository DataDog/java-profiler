---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-04 00:04:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 57 |
| CPU Cores (end) | 43 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 134 |
| Sample Rate | 2.23/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 43-57 cores)</summary>

```
1796360479 57
1796360484 57
1796360489 57
1796360494 47
1796360499 47
1796360504 47
1796360509 47
1796360514 47
1796360519 47
1796360524 47
1796360529 47
1796360534 43
1796360539 43
1796360544 43
1796360549 43
1796360554 43
1796360559 43
1796360564 43
1796360569 43
1796360574 43
```
</details>

---

