---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 12:15:59 EST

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
| CPU Cores (start) | 76 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 68 |
| Sample Rate | 1.13/sec |
| Health Score | 71% |
| Threads | 10 |
| Allocations | 38 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 11 |
| Sample Rate | 0.18/sec |
| Health Score | 11% |
| Threads | 7 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 73-85 cores)</summary>

```
1797435728 76
1797435733 76
1797435738 76
1797435743 76
1797435748 76
1797435753 76
1797435758 76
1797435763 76
1797435768 76
1797435773 76
1797435778 76
1797435783 76
1797435788 76
1797435793 85
1797435798 85
1797435803 73
1797435808 73
1797435813 73
1797435818 73
1797435823 73
```
</details>

---

