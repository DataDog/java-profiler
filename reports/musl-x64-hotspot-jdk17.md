---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 10:07:22 EST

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
| CPU Cores (start) | 80 |
| CPU Cores (end) | 86 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 116 |
| Sample Rate | 1.93/sec |
| Health Score | 121% |
| Threads | 11 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 29 |

<details>
<summary>CPU Timeline (5 unique values: 80-86 cores)</summary>

```
1797519750 80
1797519755 80
1797519760 80
1797519765 83
1797519770 83
1797519775 83
1797519780 83
1797519785 83
1797519790 83
1797519795 85
1797519800 85
1797519805 86
1797519810 86
1797519815 86
1797519820 86
1797519825 86
1797519830 84
1797519835 84
1797519840 84
1797519845 84
```
</details>

---

