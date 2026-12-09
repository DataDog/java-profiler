---
layout: default
title: musl-x64-hotspot-jdk17
---

## musl-x64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-09 05:51:32 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-x64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 91 |
| CPU Cores (end) | 59 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 110 |
| Sample Rate | 1.83/sec |
| Health Score | 114% |
| Threads | 9 |
| Allocations | 67 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 15 |
| Sample Rate | 0.25/sec |
| Health Score | 16% |
| Threads | 7 |
| Allocations | 21 |

<details>
<summary>CPU Timeline (4 unique values: 59-91 cores)</summary>

```
1796813216 91
1796813221 91
1796813226 91
1796813231 91
1796813236 91
1796813241 91
1796813246 91
1796813251 91
1796813256 91
1796813261 91
1796813266 91
1796813271 91
1796813276 91
1796813281 91
1796813286 91
1796813291 89
1796813296 89
1796813301 89
1796813306 89
1796813311 89
```
</details>

---

