---
layout: default
title: musl-x64-hotspot-jdk11
---

## musl-x64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-09 00:06:38 EST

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
| CPU Cores (start) | 32 |
| CPU Cores (end) | 32 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 127 |
| Sample Rate | 2.12/sec |
| Health Score | 132% |
| Threads | 10 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 12 |
| Allocations | 5 |

<details>
<summary>CPU Timeline (1 unique values: 32-32 cores)</summary>

```
1796792521 32
1796792526 32
1796792531 32
1796792536 32
1796792541 32
1796792546 32
1796792551 32
1796792556 32
1796792561 32
1796792566 32
1796792571 32
1796792576 32
1796792581 32
1796792586 32
1796792591 32
1796792596 32
1796792601 32
1796792606 32
1796792612 32
1796792617 32
```
</details>

---

