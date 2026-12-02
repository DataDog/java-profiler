---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-02 16:13:10 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk11 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 41 |
| CPU Cores (end) | 46 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 92 |
| Sample Rate | 1.53/sec |
| Health Score | 96% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 23 |
| Sample Rate | 0.38/sec |
| Health Score | 24% |
| Threads | 5 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 41-64 cores)</summary>

```
1796245632 41
1796245637 41
1796245642 41
1796245647 41
1796245652 41
1796245657 41
1796245662 41
1796245667 46
1796245672 46
1796245677 46
1796245682 46
1796245687 46
1796245692 46
1796245697 46
1796245702 46
1796245707 46
1796245712 46
1796245717 46
1796245722 64
1796245727 64
```
</details>

---

