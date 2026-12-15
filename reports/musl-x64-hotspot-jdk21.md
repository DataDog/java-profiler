---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 22:08:26 EST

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
| CPU Cores (start) | 94 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 113 |
| Sample Rate | 1.88/sec |
| Health Score | 117% |
| Threads | 9 |
| Allocations | 70 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 8 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (2 unique values: 94-96 cores)</summary>

```
1797303854 94
1797303859 94
1797303864 94
1797303869 94
1797303874 94
1797303879 94
1797303884 94
1797303889 96
1797303894 96
1797303899 96
1797303904 96
1797303909 96
1797303914 96
1797303919 96
1797303924 96
1797303929 96
1797303934 96
1797303939 96
1797303944 96
1797303949 96
```
</details>

---

