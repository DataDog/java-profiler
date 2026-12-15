---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 09:56:19 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 18 |
| CPU Cores (end) | 29 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 72 |
| Sample Rate | 1.20/sec |
| Health Score | 75% |
| Threads | 11 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 12 |
| Sample Rate | 0.20/sec |
| Health Score | 12% |
| Threads | 8 |
| Allocations | 14 |

<details>
<summary>CPU Timeline (4 unique values: 18-29 cores)</summary>

```
1797346287 18
1797346292 18
1797346297 18
1797346302 18
1797346307 18
1797346312 18
1797346317 18
1797346322 18
1797346327 18
1797346332 18
1797346337 18
1797346342 18
1797346347 18
1797346352 18
1797346357 18
1797346362 22
1797346367 22
1797346372 27
1797346377 27
1797346382 27
```
</details>

---

