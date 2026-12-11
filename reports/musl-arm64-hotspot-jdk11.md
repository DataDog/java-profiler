---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-11 04:25:24 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk11 |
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
| CPU Samples | 102 |
| Sample Rate | 1.70/sec |
| Health Score | 106% |
| Threads | 12 |
| Allocations | 61 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1796980788 30
1796980793 30
1796980798 30
1796980803 30
1796980808 30
1796980813 30
1796980818 30
1796980823 30
1796980828 30
1796980833 30
1796980838 30
1796980843 30
1796980848 30
1796980853 30
1796980858 30
1796980863 30
1796980868 30
1796980873 30
1796980878 30
1796980883 30
```
</details>

---

