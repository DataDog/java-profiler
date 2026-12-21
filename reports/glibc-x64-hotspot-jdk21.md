---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-21 07:22:23 EST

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
| CPU Cores (start) | 67 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 9 |
| Allocations | 17 |

<details>
<summary>CPU Timeline (4 unique values: 67-96 cores)</summary>

```
1797855467 67
1797855472 67
1797855477 67
1797855482 67
1797855487 67
1797855492 75
1797855497 75
1797855502 75
1797855507 75
1797855512 75
1797855517 75
1797855522 75
1797855527 75
1797855532 75
1797855537 75
1797855542 75
1797855547 75
1797855552 75
1797855557 75
1797855562 96
```
</details>

---

