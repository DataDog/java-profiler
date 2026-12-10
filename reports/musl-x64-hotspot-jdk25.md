---
layout: default
title: musl-x64-hotspot-jdk25
---

## musl-x64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 14:07:17 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 96 |
| CPU Cores (end) | 85 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 12 |
| Allocations | 75 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 16 |
| Sample Rate | 0.27/sec |
| Health Score | 17% |
| Threads | 9 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (3 unique values: 85-96 cores)</summary>

```
1796929352 96
1796929357 96
1796929362 96
1796929367 96
1796929372 96
1796929377 96
1796929382 96
1796929387 96
1796929392 96
1796929397 96
1796929402 96
1796929407 96
1796929412 96
1796929417 96
1796929422 96
1796929427 87
1796929432 87
1796929437 87
1796929442 87
1796929447 87
```
</details>

---

