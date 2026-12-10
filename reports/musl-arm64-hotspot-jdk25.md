---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 13:00:26 EST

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
| CPU Cores (end) | 25 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 104 |
| Sample Rate | 1.73/sec |
| Health Score | 108% |
| Threads | 12 |
| Allocations | 73 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 10 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 25-25 cores)</summary>

```
1796925372 25
1796925377 25
1796925382 25
1796925387 25
1796925392 25
1796925397 25
1796925402 25
1796925407 25
1796925412 25
1796925417 25
1796925422 25
1796925427 25
1796925432 25
1796925437 25
1796925442 25
1796925447 25
1796925452 25
1796925457 25
1796925462 25
1796925467 25
```
</details>

---

