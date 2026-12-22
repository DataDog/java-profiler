---
layout: default
title: glibc-x64-zing-jdk17
---

## glibc-x64-zing-jdk17 - ✅ PASS

**Date:** 2026-12-22 08:23:15 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | zing |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 43 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 7 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (3 unique values: 43-52 cores)</summary>

```
1797945564 43
1797945569 43
1797945574 52
1797945579 52
1797945584 52
1797945589 43
1797945594 43
1797945599 43
1797945604 43
1797945609 43
1797945614 43
1797945619 43
1797945624 43
1797945629 43
1797945634 43
1797945639 43
1797945644 43
1797945649 46
1797945654 46
1797945659 46
```
</details>

---

