---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-17 01:30:48 EST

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
| CPU Cores (start) | 23 |
| CPU Cores (end) | 37 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 146 |
| Sample Rate | 2.43/sec |
| Health Score | 152% |
| Threads | 12 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 24 |
| Sample Rate | 0.40/sec |
| Health Score | 25% |
| Threads | 9 |
| Allocations | 7 |

<details>
<summary>CPU Timeline (4 unique values: 23-51 cores)</summary>

```
1797488798 23
1797488803 23
1797488808 23
1797488813 23
1797488818 23
1797488823 25
1797488828 25
1797488833 25
1797488838 25
1797488843 25
1797488848 25
1797488853 25
1797488858 25
1797488863 25
1797488868 25
1797488873 25
1797488878 25
1797488883 25
1797488888 25
1797488893 51
```
</details>

---

