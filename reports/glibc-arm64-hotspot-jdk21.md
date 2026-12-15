---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 11:16:36 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 32 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 81 |
| Sample Rate | 1.35/sec |
| Health Score | 84% |
| Threads | 8 |
| Allocations | 76 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 6 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (4 unique values: 27-64 cores)</summary>

```
1797351166 32
1797351171 32
1797351176 32
1797351181 32
1797351186 32
1797351191 27
1797351196 27
1797351201 27
1797351206 27
1797351211 27
1797351216 27
1797351221 27
1797351226 27
1797351231 27
1797351236 27
1797351241 59
1797351246 59
1797351251 59
1797351256 59
1797351261 64
```
</details>

---

