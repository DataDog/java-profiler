---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-31 00:04:03 EST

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
| CPU Cores (start) | 30 |
| CPU Cores (end) | 30 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 101 |
| Sample Rate | 1.68/sec |
| Health Score | 105% |
| Threads | 10 |
| Allocations | 53 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 37 |
| Sample Rate | 0.62/sec |
| Health Score | 39% |
| Threads | 11 |
| Allocations | 20 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1798693183 30
1798693188 30
1798693193 30
1798693198 30
1798693203 30
1798693208 30
1798693213 30
1798693218 30
1798693223 30
1798693228 30
1798693233 30
1798693238 30
1798693243 30
1798693248 30
1798693253 30
1798693258 30
1798693263 30
1798693268 30
1798693273 30
1798693278 30
```
</details>

---

