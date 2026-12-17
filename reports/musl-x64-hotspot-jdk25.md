---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 21:20:05 EST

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
| CPU Cores (start) | 68 |
| CPU Cores (end) | 79 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 66 |
| Sample Rate | 1.10/sec |
| Health Score | 69% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 10 |
| Sample Rate | 0.17/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (2 unique values: 68-79 cores)</summary>

```
1797473756 68
1797473761 68
1797473766 68
1797473771 68
1797473776 68
1797473781 68
1797473786 68
1797473791 68
1797473796 68
1797473801 68
1797473806 68
1797473811 79
1797473816 79
1797473821 79
1797473826 79
1797473831 79
1797473836 79
1797473841 79
1797473846 79
1797473851 79
```
</details>

---

