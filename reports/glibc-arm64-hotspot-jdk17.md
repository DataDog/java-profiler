---
layout: default
title: glibc-arm64-hotspot-jdk17
---

## glibc-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 08:16:50 EST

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
| CPU Cores (start) | 36 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 75 |
| Sample Rate | 1.25/sec |
| Health Score | 78% |
| Threads | 9 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 5 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (4 unique values: 36-64 cores)</summary>

```
1797340227 36
1797340232 36
1797340237 36
1797340242 36
1797340247 36
1797340252 36
1797340257 36
1797340262 36
1797340267 36
1797340272 36
1797340277 36
1797340282 36
1797340287 36
1797340292 36
1797340297 36
1797340302 36
1797340307 36
1797340312 41
1797340317 41
1797340322 59
```
</details>

---

