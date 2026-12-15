---
layout: default
title: musl-arm64-hotspot-jdk17
---

## musl-arm64-hotspot-jdk17 - ✅ PASS

**Date:** 2026-12-15 15:13:37 EST

### Configuration
| Setting | Value |
|---------|-------|
| Platform | musl-arm64 |
| JVM | hotspot |
| Java | jdk17 |
| Container | false |

### System Diagnostics
| Metric | Value |
|--------|-------|
| CPU Cores (start) | 59 |
| CPU Cores (end) | 62 |
| Throttling | 0% |

### Test Results

#### Scenario 1: Profiler-Only ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 54 |
| Sample Rate | 0.90/sec |
| Health Score | 56% |
| Threads | 11 |
| Allocations | 63 |

#### Scenario 2: Tracer+Profiler ✅
| Metric | Value |
|--------|-------|
| Status | PASS |
| CPU Samples | 9 |
| Sample Rate | 0.15/sec |
| Health Score | 9% |
| Threads | 6 |
| Allocations | 1 |

<details>
<summary>CPU Timeline (3 unique values: 59-64 cores)</summary>

```
1797365142 59
1797365147 59
1797365152 59
1797365157 59
1797365162 59
1797365167 64
1797365172 64
1797365177 64
1797365182 64
1797365187 64
1797365192 64
1797365197 64
1797365202 64
1797365207 64
1797365212 64
1797365217 64
1797365222 64
1797365227 64
1797365232 64
1797365238 64
```
</details>

---

