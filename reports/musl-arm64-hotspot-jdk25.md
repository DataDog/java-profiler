---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-09 11:26:14 EST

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
| CPU Cores (start) | 54 |
| CPU Cores (end) | 34 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 69 |
| Sample Rate | 1.15/sec |
| Health Score | 72% |
| Threads | 8 |
| Allocations | 66 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 17 |
| Sample Rate | 0.28/sec |
| Health Score | 18% |
| Threads | 8 |
| Allocations | 19 |

<details>
<summary>CPU Timeline (4 unique values: 29-59 cores)</summary>

```
1796833178 54
1796833183 54
1796833188 54
1796833193 54
1796833198 54
1796833203 54
1796833208 54
1796833213 54
1796833218 54
1796833223 54
1796833228 54
1796833233 54
1796833238 54
1796833243 54
1796833248 54
1796833253 54
1796833258 59
1796833263 59
1796833268 59
1796833273 59
```
</details>

---

