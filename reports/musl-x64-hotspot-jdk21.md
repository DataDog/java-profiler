---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-17 07:27:05 EST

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
| CPU Cores (start) | 77 |
| CPU Cores (end) | 75 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 126 |
| Sample Rate | 2.10/sec |
| Health Score | 131% |
| Threads | 9 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 21 |
| Sample Rate | 0.35/sec |
| Health Score | 22% |
| Threads | 7 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (3 unique values: 73-77 cores)</summary>

```
1797510192 77
1797510197 77
1797510202 77
1797510207 77
1797510212 77
1797510217 77
1797510222 77
1797510227 77
1797510232 77
1797510237 77
1797510242 77
1797510247 77
1797510252 75
1797510257 75
1797510262 75
1797510267 75
1797510272 75
1797510277 75
1797510282 73
1797510287 73
```
</details>

---

