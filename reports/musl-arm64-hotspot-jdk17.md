---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-17 08:09:11 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 84 |
| Sample Rate | 1.40/sec |
| Health Score | 87% |
| Threads | 10 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 5 |
| Allocations | 13 |

<details>
<summary>CPU Timeline (2 unique values: 54-59 cores)</summary>

```
1797512696 54
1797512701 54
1797512706 54
1797512711 54
1797512716 54
1797512721 54
1797512726 54
1797512731 54
1797512736 54
1797512741 54
1797512746 54
1797512751 59
1797512756 59
1797512761 59
1797512766 59
1797512771 59
1797512776 59
1797512781 59
1797512786 59
1797512791 59
```
</details>

---

