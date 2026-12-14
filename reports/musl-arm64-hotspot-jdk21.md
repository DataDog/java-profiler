---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-14 12:01:26 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk21 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 6 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1797267337 64
1797267342 64
1797267347 64
1797267352 64
1797267357 64
1797267362 64
1797267367 64
1797267372 64
1797267377 64
1797267382 64
1797267387 64
1797267392 64
1797267397 64
1797267402 64
1797267407 64
1797267412 64
1797267417 46
1797267422 46
1797267427 46
1797267432 46
```
</details>

---

