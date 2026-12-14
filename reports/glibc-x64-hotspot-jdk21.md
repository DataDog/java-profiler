---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 09:04:12 EST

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
| CPU Cores (start) | 73 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 135 |
| Sample Rate | 2.25/sec |
| Health Score | 141% |
| Threads | 11 |
| Allocations | 74 |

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
<summary>CPU Timeline (4 unique values: 69-75 cores)</summary>

```
1797256687 73
1797256692 73
1797256697 73
1797256702 73
1797256707 73
1797256712 73
1797256717 73
1797256722 73
1797256727 73
1797256732 73
1797256737 73
1797256742 75
1797256747 75
1797256752 75
1797256757 69
1797256762 69
1797256767 69
1797256772 69
1797256777 69
1797256782 69
```
</details>

---

