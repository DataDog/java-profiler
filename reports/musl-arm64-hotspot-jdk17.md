---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-11 15:39:20 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 25 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 85 |
| Sample Rate | 1.42/sec |
| Health Score | 89% |
| Threads | 9 |
| Allocations | 49 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 6 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (2 unique values: 25-30 cores)</summary>

```
1797021264 25
1797021269 25
1797021274 25
1797021279 25
1797021284 25
1797021289 25
1797021294 25
1797021299 30
1797021304 30
1797021309 30
1797021314 30
1797021319 30
1797021324 30
1797021329 30
1797021334 30
1797021339 30
1797021344 30
1797021349 30
1797021354 30
1797021359 30
```
</details>

---

