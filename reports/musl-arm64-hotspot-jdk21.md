---
layout: default
title: musl-arm64-hotspot-jdk21
---

## musl-arm64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-09 00:06:38 EST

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
| CPU Cores (start) | 48 |
| CPU Cores (end) | 18 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 74 |
| Sample Rate | 1.23/sec |
| Health Score | 77% |
| Threads | 9 |
| Allocations | 80 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 14 |
| Sample Rate | 0.23/sec |
| Health Score | 14% |
| Threads | 5 |
| Allocations | 24 |

<details>
<summary>CPU Timeline (2 unique values: 18-48 cores)</summary>

```
1796792531 48
1796792536 18
1796792541 18
1796792546 18
1796792551 18
1796792556 18
1796792561 18
1796792566 18
1796792571 18
1796792576 18
1796792581 18
1796792586 18
1796792591 18
1796792596 18
1796792601 18
1796792606 18
1796792611 18
1796792616 18
1796792621 18
1796792627 18
```
</details>

---

