---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-18 09:29:35 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 8 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 9 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797603921 30
1797603926 30
1797603931 30
1797603936 30
1797603941 30
1797603946 30
1797603951 30
1797603956 30
1797603961 30
1797603966 30
1797603971 30
1797603976 30
1797603982 30
1797603987 30
1797603992 30
1797603997 30
1797604002 30
1797604007 30
1797604012 30
1797604017 30
```
</details>

---

