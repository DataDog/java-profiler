---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 05:55:32 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 10 |
| Allocations | 55 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 8 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797504617 30
1797504622 30
1797504627 30
1797504632 30
1797504637 30
1797504642 30
1797504647 30
1797504652 30
1797504657 30
1797504662 30
1797504667 30
1797504672 30
1797504677 30
1797504682 30
1797504687 30
1797504692 30
1797504697 30
1797504702 30
1797504707 30
1797504712 30
```
</details>

---

