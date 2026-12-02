---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 09:27:49 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk11 |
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
| CPU Samples | 133 |
| Sample Rate | 2.22/sec |
| Health Score | 139% |
| Threads | 10 |
| Allocations | 54 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 9 |
| Allocations | 2 |

<details>
<summary>CPU Timeline (3 unique values: 59-66 cores)</summary>

```
1796221359 64
1796221364 64
1796221369 64
1796221374 64
1796221379 64
1796221384 64
1796221389 64
1796221394 64
1796221399 64
1796221404 64
1796221409 64
1796221414 64
1796221419 64
1796221424 64
1796221429 64
1796221434 64
1796221439 64
1796221444 66
1796221449 66
1796221454 66
```
</details>

---

