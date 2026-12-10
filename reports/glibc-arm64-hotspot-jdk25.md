---
layout: default
title: glibc-arm64-hotspot-jdk25
---

## glibc-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-10 07:43:58 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | glibc-arm64 |
| JVM | hotspot |
| Java | jdk25 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 64 |
| CPU Cores (end) | 54 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 87 |
| Sample Rate | 1.45/sec |
| Health Score | 91% |
| Threads | 10 |
| Allocations | 57 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 25 |
| Sample Rate | 0.42/sec |
| Health Score | 26% |
| Threads | 11 |
| Allocations | 27 |

<details>
<summary>CPU Timeline (2 unique values: 54-64 cores)</summary>

```
1796906202 64
1796906207 64
1796906212 64
1796906217 64
1796906222 64
1796906227 64
1796906232 64
1796906237 64
1796906242 64
1796906247 64
1796906252 64
1796906257 64
1796906262 64
1796906267 64
1796906272 54
1796906277 54
1796906282 54
1796906287 54
1796906292 54
1796906297 54
```
</details>

---

