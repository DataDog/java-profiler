---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-16 15:20:16 EST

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
| CPU Cores (start) | 64 |
| CPU Cores (end) | 64 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 114 |
| Sample Rate | 1.90/sec |
| Health Score | 119% |
| Threads | 12 |
| Allocations | 85 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 42 |
| Sample Rate | 0.70/sec |
| Health Score | 44% |
| Threads | 13 |
| Allocations | 25 |

<details>
<summary>CPU Timeline (1 unique values: 64-64 cores)</summary>

```
1797452123 64
1797452128 64
1797452133 64
1797452138 64
1797452143 64
1797452148 64
1797452153 64
1797452158 64
1797452163 64
1797452168 64
1797452173 64
1797452178 64
1797452183 64
1797452188 64
1797452193 64
1797452198 64
1797452203 64
1797452208 64
1797452213 64
1797452218 64
```
</details>

---

