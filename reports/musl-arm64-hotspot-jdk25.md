---
layout: default
title: musl-arm64-hotspot-jdk25
---

## musl-arm64-hotspot-jdk25 - ✅ PASS

**Date:** 2026-12-07 06:53:00 EST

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
| CPU Cores (start) | 19 |
| CPU Cores (end) | 31 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 83 |
| Sample Rate | 1.38/sec |
| Health Score | 86% |
| Threads | 7 |
| Allocations | 58 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 18 |
| Sample Rate | 0.30/sec |
| Health Score | 19% |
| Threads | 6 |
| Allocations | 18 |

<details>
<summary>CPU Timeline (3 unique values: 19-36 cores)</summary>

```
1796644157 19
1796644162 19
1796644167 19
1796644172 19
1796644177 19
1796644182 19
1796644187 19
1796644192 19
1796644197 19
1796644202 19
1796644207 19
1796644212 19
1796644217 19
1796644222 19
1796644227 19
1796644232 31
1796644237 31
1796644242 31
1796644247 31
1796644252 31
```
</details>

---

