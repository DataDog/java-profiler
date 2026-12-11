---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 12:10:43 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 76 |
| CPU Cores (end) | 71 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 174 |
| Sample Rate | 2.90/sec |
| Health Score | 181% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 34 |
| Sample Rate | 0.57/sec |
| Health Score | 36% |
| Threads | 8 |
| Allocations | 10 |

<details>
<summary>CPU Timeline (6 unique values: 71-79 cores)</summary>

```
1797008767 76
1797008772 76
1797008777 76
1797008782 76
1797008787 76
1797008792 76
1797008797 74
1797008802 74
1797008807 74
1797008812 74
1797008817 74
1797008822 74
1797008827 74
1797008832 74
1797008837 74
1797008842 74
1797008847 74
1797008852 72
1797008857 72
1797008862 72
```
</details>

---

