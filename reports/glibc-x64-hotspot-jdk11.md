---
layout: default
title: glibc-x64-hotspot-jdk11
---

## glibc-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-14 12:01:25 EST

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
| CPU Cores (start) | 51 |
| CPU Cores (end) | 96 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 125 |
| Sample Rate | 2.08/sec |
| Health Score | 130% |
| Threads | 8 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 4 |

<details>
<summary>CPU Timeline (3 unique values: 51-96 cores)</summary>

```
1797267385 51
1797267390 51
1797267395 51
1797267400 51
1797267405 51
1797267410 51
1797267415 51
1797267420 68
1797267425 68
1797267430 68
1797267435 68
1797267440 68
1797267445 68
1797267450 68
1797267455 68
1797267460 96
1797267465 96
1797267470 96
1797267475 96
1797267480 96
```
</details>

---

