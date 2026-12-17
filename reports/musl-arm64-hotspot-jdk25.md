---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-17 09:44:00 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk25 |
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
| CPU Samples | 82 |
| Sample Rate | 1.37/sec |
| Health Score | 86% |
| Threads | 10 |
| Allocations | 56 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 8 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 20-30 cores)</summary>

```
1797518352 25
1797518357 25
1797518362 25
1797518367 25
1797518372 25
1797518377 25
1797518382 25
1797518387 25
1797518392 25
1797518397 20
1797518402 20
1797518407 20
1797518412 20
1797518417 20
1797518422 20
1797518427 20
1797518433 20
1797518438 20
1797518443 20
1797518448 20
```
</details>

---

