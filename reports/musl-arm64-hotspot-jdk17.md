---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 09:04:28 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 35 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 90 |
| Sample Rate | 1.50/sec |
| Health Score | 94% |
| Threads | 9 |
| Allocations | 62 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 30-35 cores)</summary>

```
1796824783 30
1796824788 30
1796824793 30
1796824798 30
1796824803 30
1796824808 30
1796824813 30
1796824818 30
1796824823 35
1796824828 35
1796824833 35
1796824838 35
1796824843 35
1796824848 35
1796824853 35
1796824858 35
1796824863 35
1796824868 35
1796824873 35
1796824878 35
```
</details>

---

