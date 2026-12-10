---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-10 13:38:05 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 83 |
| CPU Cores (end) | 87 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 147 |
| Sample Rate | 2.45/sec |
| Health Score | 153% |
| Threads | 14 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 11 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (2 unique values: 83-87 cores)</summary>

```
1796927592 83
1796927597 83
1796927602 83
1796927607 83
1796927612 83
1796927617 87
1796927622 87
1796927627 87
1796927632 87
1796927637 87
1796927642 87
1796927647 87
1796927652 87
1796927657 87
1796927662 87
1796927667 87
1796927672 87
1796927677 87
1796927682 87
1796927687 87
```
</details>

---

