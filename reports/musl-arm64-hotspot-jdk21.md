---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 10:23:10 EST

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
| CPU Cores (start) | 29 |
| CPU Cores (end) | 45 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 93 |
| Sample Rate | 1.55/sec |
| Health Score | 97% |
| Threads | 11 |
| Allocations | 77 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 30 |
| Sample Rate | 0.50/sec |
| Health Score | 31% |
| Threads | 11 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (4 unique values: 27-45 cores)</summary>

```
1796829516 29
1796829521 29
1796829526 29
1796829531 29
1796829536 29
1796829541 29
1796829546 29
1796829551 29
1796829556 29
1796829561 29
1796829566 29
1796829571 29
1796829576 29
1796829581 29
1796829586 27
1796829591 27
1796829596 27
1796829601 27
1796829606 27
1796829611 27
```
</details>

---

