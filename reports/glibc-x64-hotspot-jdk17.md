---
layout: default
title: glibc-x64-hotspot-jdk17
---

## glibc-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 12:37:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 61 |
| CPU Cores (end) | 70 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 119 |
| Sample Rate | 1.98/sec |
| Health Score | 124% |
| Threads | 11 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 5 |
| Allocations | 12 |

<details>
<summary>CPU Timeline (4 unique values: 59-70 cores)</summary>

```
1797269569 61
1797269574 61
1797269579 61
1797269584 61
1797269589 61
1797269594 61
1797269599 61
1797269604 61
1797269609 61
1797269614 61
1797269619 61
1797269624 61
1797269629 59
1797269634 59
1797269639 68
1797269644 68
1797269649 68
1797269654 68
1797269659 68
1797269664 70
```
</details>

---

