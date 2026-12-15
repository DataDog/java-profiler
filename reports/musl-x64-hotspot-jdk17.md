---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 12:15:23 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 26 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 132 |
| Sample Rate | 2.20/sec |
| Health Score | 138% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (4 unique values: 23-46 cores)</summary>

```
1797354614 26
1797354619 24
1797354624 24
1797354629 24
1797354634 24
1797354639 24
1797354644 24
1797354649 24
1797354654 24
1797354659 26
1797354664 26
1797354669 23
1797354674 23
1797354679 23
1797354684 23
1797354689 23
1797354694 23
1797354699 23
1797354704 23
1797354709 26
```
</details>

---

