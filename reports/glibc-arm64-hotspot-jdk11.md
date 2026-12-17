---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 19:42:39 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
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
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 9 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1797467946 32
1797467951 32
1797467956 32
1797467961 32
1797467966 32
1797467971 32
1797467976 32
1797467981 32
1797467986 32
1797467991 32
1797467996 32
1797468001 32
1797468006 32
1797468011 32
1797468016 32
1797468021 32
1797468026 32
1797468031 32
1797468036 32
1797468041 32
```
</details>

---

