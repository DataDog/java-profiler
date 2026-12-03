---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-03 12:24:24 EST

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
| CPU Cores (start) | 33 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 121 |
| Sample Rate | 2.02/sec |
| Health Score | 126% |
| Threads | 10 |
| Allocations | 72 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 6 |

<details>
<summary>CPU Timeline (2 unique values: 33-35 cores)</summary>

```
1796318359 33
1796318364 33
1796318369 35
1796318374 35
1796318379 35
1796318384 35
1796318389 35
1796318394 35
1796318399 35
1796318404 35
1796318409 35
1796318414 35
1796318419 35
1796318424 35
1796318429 35
1796318434 35
1796318439 35
1796318444 35
1796318449 35
1796318454 35
```
</details>

---

