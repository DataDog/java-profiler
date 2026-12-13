---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-13 05:51:49 EST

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
| CPU Cores (start) | 33 |
| CPU Cores (end) | 77 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 60 |
| Sample Rate | 1.00/sec |
| Health Score | 62% |
| Threads | 9 |
| Allocations | 65 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 8 |
| Sample Rate | 0.13/sec |
| Health Score | 8% |
| Threads | 5 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (3 unique values: 33-77 cores)</summary>

```
1797158788 33
1797158793 33
1797158798 33
1797158803 68
1797158808 68
1797158813 77
1797158818 77
1797158823 77
1797158828 77
1797158833 77
1797158838 77
1797158844 77
1797158849 77
1797158854 77
1797158859 77
1797158864 77
1797158869 77
1797158874 77
1797158879 77
1797158884 77
```
</details>

---

