---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-27 00:05:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 89 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 64 |
| Sample Rate | 1.07/sec |
| Health Score | 67% |
| Threads | 9 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 10 |
| Allocations | 11 |

<details>
<summary>CPU Timeline (4 unique values: 89-96 cores)</summary>

```
1798347683 89
1798347688 89
1798347693 89
1798347698 89
1798347703 89
1798347708 89
1798347713 89
1798347718 89
1798347723 89
1798347728 92
1798347733 92
1798347738 92
1798347743 92
1798347748 94
1798347753 94
1798347758 94
1798347763 94
1798347768 94
1798347773 94
1798347778 94
```
</details>

---

