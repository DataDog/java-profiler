---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 23:12:55 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797480568 30
1797480573 30
1797480578 30
1797480583 30
1797480588 30
1797480593 30
1797480598 30
1797480603 30
1797480608 30
1797480613 30
1797480618 30
1797480623 30
1797480628 30
1797480633 30
1797480638 30
1797480643 30
1797480648 30
1797480653 30
1797480658 30
1797480663 30
```
</details>

---

