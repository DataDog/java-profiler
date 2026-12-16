---
layout: default
title: glibc-x64-hotspot-jdk25
---

## glibc-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-16 14:41:35 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 11 |
| Allocations | 43 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 6 |
| Allocations | 3 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797449778 32
1797449783 32
1797449788 32
1797449793 32
1797449798 32
1797449803 32
1797449808 32
1797449813 32
1797449818 32
1797449823 32
1797449828 32
1797449833 32
1797449838 32
1797449843 32
1797449848 32
1797449853 32
1797449858 32
1797449863 32
1797449868 32
1797449873 32
```
</details>

---

