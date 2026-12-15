---
layout: default
title: glibc-arm64-hotspot-jdk21
---

## glibc-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 08:16:50 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 78 |
| Sample Rate | 1.30/sec |
| Health Score | 81% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (3 unique values: 54-64 cores)</summary>

```
1797340283 64
1797340288 64
1797340293 64
1797340298 59
1797340303 59
1797340308 59
1797340313 59
1797340318 59
1797340323 59
1797340328 59
1797340333 59
1797340338 54
1797340343 54
1797340348 54
1797340353 54
1797340358 54
1797340363 54
1797340368 54
1797340373 54
1797340378 54
```
</details>

---

