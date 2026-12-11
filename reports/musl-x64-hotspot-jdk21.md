---
layout: default
title: musl-x64-hotspot-jdk21
---

## musl-x64-hotspot-jdk21 - ✅ PASS

**Date:** 2026-12-11 05:54:13 EST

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
| CPU Cores (start) | 72 |
| CPU Cores (end) | 67 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 128 |
| Sample Rate | 2.13/sec |
| Health Score | 133% |
| Threads | 10 |
| Allocations | 64 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 20 |
| Sample Rate | 0.33/sec |
| Health Score | 21% |
| Threads | 9 |
| Allocations | 8 |

<details>
<summary>CPU Timeline (6 unique values: 67-80 cores)</summary>

```
1796986191 72
1796986196 80
1796986201 80
1796986206 80
1796986211 80
1796986216 80
1796986221 80
1796986226 80
1796986231 80
1796986236 80
1796986241 80
1796986246 80
1796986251 76
1796986256 76
1796986261 78
1796986266 78
1796986271 78
1796986276 78
1796986281 69
1796986286 69
```
</details>

---

