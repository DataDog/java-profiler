---
layout: default
title: glibc-arm64-hotspot-jdk11
---

## glibc-arm64-hotspot-jdk11 - ✅ PASS

**Date:** 2026-12-15 07:56:13 EST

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
| CPU Samples | 91 |
| Sample Rate | 1.52/sec |
| Health Score | 95% |
| Threads | 9 |
| Allocations | 60 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 26 |
| Sample Rate | 0.43/sec |
| Health Score | 27% |
| Threads | 9 |
| Allocations | 15 |

<details>
<summary>CPU Timeline (1 unique values: 30-30 cores)</summary>

```
1797339159 30
1797339164 30
1797339169 30
1797339174 30
1797339179 30
1797339184 30
1797339189 30
1797339194 30
1797339199 30
1797339204 30
1797339209 30
1797339214 30
1797339219 30
1797339224 30
1797339229 30
1797339234 30
1797339239 30
1797339244 30
1797339249 30
1797339254 30
```
</details>

---

