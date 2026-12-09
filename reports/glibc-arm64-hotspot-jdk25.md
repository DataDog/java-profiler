---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 16:31:29 EST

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
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 9 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 7 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (3 unique values: 30-64 cores)</summary>

```
1796851583 30
1796851588 30
1796851593 30
1796851598 30
1796851603 60
1796851608 60
1796851613 60
1796851618 60
1796851623 60
1796851628 60
1796851633 60
1796851638 60
1796851643 64
1796851648 64
1796851653 64
1796851658 64
1796851663 64
1796851668 64
1796851673 64
1796851678 64
```
</details>

---

