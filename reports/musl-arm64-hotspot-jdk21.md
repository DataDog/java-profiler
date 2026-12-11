---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 12:18:46 EST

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
| CPU Cores (start) | 36 |
| CPU Cores (end) | 41 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 88 |
| Sample Rate | 1.47/sec |
| Health Score | 92% |
| Threads | 11 |
| Allocations | 69 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 19 |
| Sample Rate | 0.32/sec |
| Health Score | 20% |
| Threads | 9 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 36-46 cores)</summary>

```
1797009237 36
1797009242 36
1797009247 36
1797009252 36
1797009257 36
1797009262 36
1797009267 36
1797009272 36
1797009277 41
1797009282 41
1797009287 41
1797009292 41
1797009297 41
1797009302 41
1797009307 46
1797009312 46
1797009317 41
1797009322 41
1797009327 41
1797009332 41
```
</details>

---

