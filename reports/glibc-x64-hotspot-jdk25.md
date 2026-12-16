---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 13:45:01 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 74 |
| CPU Cores (end) | 78 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 70 |
| Sample Rate | 1.17/sec |
| Health Score | 73% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 5 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 74-78 cores)</summary>

```
1797446421 74
1797446426 74
1797446431 74
1797446436 74
1797446441 74
1797446446 76
1797446451 76
1797446456 76
1797446461 76
1797446466 76
1797446471 76
1797446476 76
1797446481 76
1797446486 76
1797446491 76
1797446496 76
1797446501 76
1797446506 76
1797446511 76
1797446516 76
```
</details>

---

