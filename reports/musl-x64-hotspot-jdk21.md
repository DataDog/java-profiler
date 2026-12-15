---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-15 09:56:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 56 |
| CPU Cores (end) | 58 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 9 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 7 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (3 unique values: 56-59 cores)</summary>

```
1797346273 56
1797346278 56
1797346283 59
1797346288 59
1797346293 59
1797346298 59
1797346303 59
1797346308 59
1797346313 59
1797346318 59
1797346323 59
1797346328 59
1797346333 59
1797346338 59
1797346343 59
1797346348 59
1797346353 59
1797346358 59
1797346363 59
1797346368 59
```
</details>

---

