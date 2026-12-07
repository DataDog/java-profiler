---
layout: default
title: musl-arm64-hotspot-jdk11
---

## musl-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-07 06:53:00 EST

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
| CPU Cores (start) | 19 |
| CPU Cores (end) | 26 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 106 |
| Sample Rate | 1.77/sec |
| Health Score | 111% |
| Threads | 8 |
| Allocations | 47 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 7 |
| Allocations | 23 |

<details>
<summary>CPU Timeline (4 unique values: 19-36 cores)</summary>

```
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
1796644257 31
1796644262 31
1796644267 31
```
</details>

---

