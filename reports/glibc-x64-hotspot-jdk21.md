---
layout: default
title: glibc-x64-hotspot-jdk21
---

## glibc-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 13:54:53 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 91 |
| CPU Cores (end) | 90 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 131 |
| Sample Rate | 2.18/sec |
| Health Score | 136% |
| Threads | 12 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 7 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (4 unique values: 87-93 cores)</summary>

```
1797015018 91
1797015023 91
1797015028 91
1797015033 91
1797015038 91
1797015043 93
1797015048 93
1797015053 93
1797015058 93
1797015063 87
1797015068 87
1797015073 87
1797015078 87
1797015083 87
1797015088 87
1797015093 87
1797015098 87
1797015103 87
1797015108 87
1797015113 87
```
</details>

---

