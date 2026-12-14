---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-14 17:27:04 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 13 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 77 |
| Sample Rate | 1.28/sec |
| Health Score | 80% |
| Threads | 10 |
| Allocations | 59 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 13 |
| Sample Rate | 0.22/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 13-33 cores)</summary>

```
1797286977 13
1797286982 13
1797286987 13
1797286992 33
1797286997 33
1797287002 33
1797287007 33
1797287012 13
1797287017 13
1797287022 13
1797287027 13
1797287032 13
1797287037 13
1797287042 13
1797287047 13
1797287052 13
1797287057 13
1797287062 26
1797287067 26
1797287072 26
```
</details>

---

