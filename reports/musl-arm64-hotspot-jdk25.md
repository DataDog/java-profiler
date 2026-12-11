---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-11 04:23:40 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 96 |
| Sample Rate | 1.60/sec |
| Health Score | 100% |
| Threads | 10 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 10 |
| Allocations | 22 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796980670 30
1796980675 30
1796980680 30
1796980685 30
1796980690 30
1796980696 30
1796980701 30
1796980706 30
1796980711 30
1796980716 30
1796980721 30
1796980726 30
1796980731 30
1796980736 30
1796980741 30
1796980746 30
1796980751 30
1796980756 30
1796980761 30
1796980766 30
```
</details>

---

